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
  CALCDATA_AIR_MODEL_INPUT_MAP = 0,
  CALCDATA_AIR_MODEL_INPUT_TPS,

  CALCDATA_AIR_MODEL_INPUT_MAX
}ecu_core_calcdata_air_model_input_t;

typedef enum {
  CALCDATA_AIR_MODEL_OUTPUT_VOLUMETRIC_EFFICIENCY = 0,
  CALCDATA_AIR_MODEL_OUTPUT_MODEL,

  CALCDATA_AIR_MODEL_OUTPUT_MAX
}ecu_core_calcdata_air_model_output_t;

static error_t model_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_model(ecu_core_ctx_t *ctx, const void *userdata);

/* Priority can change independently of the execution plan. */
static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_AIR_MODEL_INPUT_MAP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_VE_MAP
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_MODEL_INPUT_TPS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_VE_TPS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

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
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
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
  const ecu_config_calcdata_setup_air_calc_model_source_t *source;

  (void)builder;
  for(uint32_t i = 0; i < ITEMSOF(setup->sources); i++) {
    source = &setup->sources[i];
    BREAK_IF(source->model == CALCDATA_AIR_CALC_MODEL_SOURCE_NONE);
    RETURN_IF(source->model != CALCDATA_AIR_CALC_MODEL_SOURCE_MAP &&
        source->model != CALCDATA_AIR_CALC_MODEL_SOURCE_TPS, E_NOTSUPPORT);
    RETURN_IF(source->iat_influence.direct_type >= CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_MAX, E_PARAM);
  }

  return E_OK;
}

static void air_model(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_value_ctx_t ve = {0};
  ecu_core_runtime_value_ctx_t model = {0};
  const ecu_config_calcdata_setup_air_calc_model_t *setup = &ctx->calibration->calcdata.setup.air_calc_model;
  ecu_config_calcdata_setup_air_calc_model_source_type_t source;
  ecu_core_calcdata_air_model_input_t input;

  for(uint32_t i = 0; i < ITEMSOF(setup->sources); i++) {
    source = setup->sources[i].model;
    if(source == CALCDATA_AIR_CALC_MODEL_SOURCE_MAP) {
      input = CALCDATA_AIR_MODEL_INPUT_MAP;
    } else if(source == CALCDATA_AIR_CALC_MODEL_SOURCE_TPS) {
      input = CALCDATA_AIR_MODEL_INPUT_TPS;
    } else {
      break;
    }
    if(step->inputs[input].value->valid) {
      ve = *step->inputs[input].value;
      model.value = source;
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
