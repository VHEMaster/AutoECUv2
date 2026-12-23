/*
 * calcdata_air_charge.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air_charge.h"
#include "Air/calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_CHARGE_INPUT_VOLUMETRIC_EFFICIENCY = 0,
  CALCDATA_AIR_CHARGE_INPUT_MODEL,

  CALCDATA_AIR_CHARGE_INPUT_MAX
}ecu_core_calcdata_air_charge_input_t;

typedef enum {
  CALCDATA_AIR_CHARGE_OUTPUT_CYCLE_CHARGE = 0,

  CALCDATA_AIR_CHARGE_OUTPUT_MAX
}ecu_core_calcdata_air_charge_output_t;

static error_t charge_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_charge(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_AIR_CHARGE_INPUT_VOLUMETRIC_EFFICIENCY] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_CHARGE_INPUT_MODEL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_AIR_CHARGE_OUTPUT_CYCLE_CHARGE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = air_charge,
    .configure = charge_configure,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_AIR_CHILD_CHARGE,
    .steps = &step_config,
    .steps_count = 1
};

static error_t charge_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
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
  const ecu_config_calcdata_setup_air_calc_model_source_t *source;

  do {
    for(uint32_t i = 0; i < ITEMSOF(setup->sources); i++) {
      source = &setup->sources[i];
      if(source->model == CALCDATA_AIR_CALC_MODEL_SOURCE_NONE) {
        break;
      }
      BREAK_IF_ACTION(source->model != CALCDATA_AIR_CALC_MODEL_SOURCE_MAP &&
          source->model != CALCDATA_AIR_CALC_MODEL_SOURCE_TPS, err = E_NOTSUPPORT);
      switch(source->iat_influence.direct_type) {
        case CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_RECALC:
          input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD;
          break;
        case CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_TABLE:
          input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_DIRECT_INFLUENCE;
          break;
        case CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_NONE:
          continue;
        default:
          err = E_PARAM;
          break;
      }
      BREAK_IF(err != E_OK);
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void air_charge(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_config_calcdata_setup_air_calc_model_t *setup = &ctx->calibration->calcdata.setup.air_calc_model;
  const ecu_core_runtime_value_ctx_t *ve = step->inputs[CALCDATA_AIR_CHARGE_INPUT_VOLUMETRIC_EFFICIENCY].value;
  const ecu_core_runtime_value_ctx_t *model = step->inputs[CALCDATA_AIR_CHARGE_INPUT_MODEL].value;
  ecu_core_runtime_value_ctx_t result = {0};
  float pressure = setup->normal_conditions.absolute_pressure;
  float density = math_calc_air_density_mgcc(setup->normal_conditions.air_temperature, pressure);
  uint32_t input = CALCDATA_AIR_CHARGE_INPUT_MAX;
  uint32_t index;
  const ecu_config_calcdata_setup_air_calc_model_source_t *source;
  const ecu_core_runtime_value_ctx_t *temperature;

  if(ve->valid && model->valid && model->value >= 0 && model->value < ITEMSOF(setup->sources)) {
    index = model->value;
    for(uint32_t i = 0; i <= index; i++) {
      source = &setup->sources[i];
      if(source->model == CALCDATA_AIR_CALC_MODEL_SOURCE_NONE) {
        break;
      }
      if(source->iat_influence.direct_type != CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_NONE) {
        temperature = step->inputs[input++].value;
        if(i == index && temperature->valid) {
          if(source->iat_influence.direct_type == CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_RECALC) {
            density = math_calc_air_density_mgcc(temperature->value, pressure);
          } else {
            density *= temperature->value;
          }
        }
      }
      if(i == index) {
        result.value = ve->value * density * (ctx->calibration->cylinders.engine_displacement / ctx->runtime.global.cylinders_count);
        result.valid = true;
      }
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_AIR_CHARGE_OUTPUT_CYCLE_CHARGE, result);
}

error_t calcdata_air_charge_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
