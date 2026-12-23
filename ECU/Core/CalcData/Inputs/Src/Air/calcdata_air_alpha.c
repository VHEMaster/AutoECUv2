/*
 * calcdata_air_alpha.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air_alpha.h"
#include "Air/calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_ALPHA_INPUT_IAT_TYPE = 0,
  CALCDATA_AIR_ALPHA_INPUT_IAT_ALPHA_CHARGE,
  CALCDATA_AIR_ALPHA_INPUT_IAT_ALPHA_MAF,

  CALCDATA_AIR_ALPHA_INPUT_MAX
}ecu_core_calcdata_air_alpha_input_t;

typedef enum {
  CALCDATA_AIR_ALPHA_OUTPUT_IAT_ALPHA_BLENDING = 0,

  CALCDATA_AIR_ALPHA_OUTPUT_MAX
}ecu_core_calcdata_air_alpha_output_t;

static void air_alpha(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_AIR_ALPHA_INPUT_IAT_TYPE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TYPE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_ALPHA_INPUT_IAT_ALPHA_CHARGE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_ALPHA_INPUT_IAT_ALPHA_MAF] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_MAF
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_AIR_ALPHA_OUTPUT_IAT_ALPHA_BLENDING] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_BLENDING
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = air_alpha,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_AIR_CHILD_ALPHA,
    .steps = &step_config,
    .steps_count = 1
};

static void air_alpha(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *type = step->inputs[CALCDATA_AIR_ALPHA_INPUT_IAT_TYPE].value;
  const ecu_core_runtime_value_ctx_t *charge = step->inputs[CALCDATA_AIR_ALPHA_INPUT_IAT_ALPHA_CHARGE].value;
  const ecu_core_runtime_value_ctx_t *maf = step->inputs[CALCDATA_AIR_ALPHA_INPUT_IAT_ALPHA_MAF].value;
  ecu_core_runtime_value_ctx_t result = {0};
  const ecu_config_calcdata_setup_iat_sensor_t *sensor;

  if(type->valid && type->value >= 0 && type->value < ECU_CONFIG_IO_IAT_MAX) {
    sensor = &ctx->calibration->calcdata.setup.iat_model.sensors[(uint32_t)type->value];
    result = sensor->alpha_blending.model == CALCDATA_IAT_MODEL_MAF ? *maf : *charge;
  }
  calcdata_step_publish(ctx, step, CALCDATA_AIR_ALPHA_OUTPUT_IAT_ALPHA_BLENDING, result);
}

error_t calcdata_air_alpha_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
