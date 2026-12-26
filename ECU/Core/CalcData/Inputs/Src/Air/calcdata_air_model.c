/*
 * calcdata_air_model.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air_model.h"
#include "Air/calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_MODEL_OUTPUT_VOLUMETRIC_EFFICIENCY = 0,
  CALCDATA_AIR_MODEL_OUTPUT_MODEL,

  CALCDATA_AIR_MODEL_OUTPUT_MAX
}ecu_core_calcdata_air_model_output_t;

static error_t model_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_model(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_AIR_MODEL_OUTPUT_VOLUMETRIC_EFFICIENCY] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY
        }
    },
    [CALCDATA_AIR_MODEL_OUTPUT_MODEL] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = air_model,
    .configure = model_configure,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_AIR_CHILD_MODEL,
    .steps = &step_config,
    .steps_count = 1
};

static error_t model_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  const ecu_config_calcdata_setup_air_calc_model_t *setup = &ctx->calibration->calcdata.setup.air_calc_model;
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_BANK,
          .bank.instance_mode = CALCDATA_INSTANCE_CURRENT_BANK
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  error_t err = E_OK;

  do {
    for(uint32_t i = 0; i < ITEMSOF(setup->sources); i++) {
      BREAK_IF(setup->sources[i].model == CALCDATA_AIR_CALC_MODEL_SOURCE_NONE);
      switch(setup->sources[i].model) {
        case CALCDATA_AIR_CALC_MODEL_SOURCE_MAP:
          input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_VE_MAP;
          break;
        case CALCDATA_AIR_CALC_MODEL_SOURCE_TPS:
          input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_VE_TPS;
          break;
        default:
          err = E_NOTSUPPORT;
          break;
      }
      BREAK_IF(err != E_OK);
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void air_model(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_value_ctx_t ve = {0};
  ecu_core_runtime_value_ctx_t model = {0};

  for(uint32_t i = 0; i < step->inputs_count; i++) {
    if(step->inputs[i].value->valid) {
      ve = *step->inputs[i].value;
      model.value = ctx->calibration->calcdata.setup.air_calc_model.sources[i].model;
      model.valid = true;
      break;
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_AIR_MODEL_OUTPUT_VOLUMETRIC_EFFICIENCY, ve);
  calcdata_step_publish(ctx, step, CALCDATA_AIR_MODEL_OUTPUT_MODEL, model);
}

error_t calcdata_air_model_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
