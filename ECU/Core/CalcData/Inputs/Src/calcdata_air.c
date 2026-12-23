/*
 * calcdata_air.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_STEP_ALPHA,
  CALCDATA_AIR_STEP_MANIFOLD,
  CALCDATA_AIR_STEP_MODEL,
  CALCDATA_AIR_STEP_CHARGE,
  CALCDATA_AIR_STEP_BANK_MAF,
  CALCDATA_AIR_STEP_TOTAL_MAF,
}ecu_core_calcdata_air_step_t;

static void air_alpha(ecu_core_ctx_t *ctx, const void *userdata);
static void air_manifold(ecu_core_ctx_t *ctx, const void *userdata);
static error_t model_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_model(ecu_core_ctx_t *ctx, const void *userdata);
static error_t charge_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_charge(ecu_core_ctx_t *ctx, const void *userdata);
static void air_bank_maf(ecu_core_ctx_t *ctx, const void *userdata);
static error_t total_maf_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_total_maf(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t air_alpha_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TYPE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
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

static const ecu_core_calcdata_parameter_ref_t air_alpha_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_BLENDING
        }
    },
};

static const ecu_core_calcdata_dependency_t air_manifold_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TEMPERATURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TYPE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_BLENDING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_DIRECT,
            .direct.bitfield = {
                .entity = ECU_COMMON_ENTITY_TIMING,
                .type = ECU_TIMING_TYPE_BASE,
                .instance = ECU_TIMING_BASE_1,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_TIMING_BASE_READ_PARAM_PERIOD
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t air_manifold_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t air_model_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY
        }
    },
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_AIR_MODEL
        }
    },
};

static const ecu_core_calcdata_dependency_t air_charge_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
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

static const ecu_core_calcdata_parameter_ref_t air_charge_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
        }
    },
};

static const ecu_core_calcdata_dependency_t air_bank_maf_dependencies[] = {
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_IO,
            .io = {
                .role = CALCDATA_IO_ROLE_CKP,
                .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t air_bank_maf_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
        }
    },
};

static const ecu_core_calcdata_parameter_ref_t air_total_maf_outputs[] = {
    {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW
    },
};

static const ecu_core_calcdata_step_t air_steps[] = {
    {
        .id = CALCDATA_AIR_STEP_ALPHA,
        .scope = CALCDATA_SCOPE_BANK,
        .process = air_alpha,
        .dependencies = air_alpha_dependencies,
        .dependencies_count = ITEMSOF(air_alpha_dependencies),
        .outputs = air_alpha_outputs,
        .outputs_count = ITEMSOF(air_alpha_outputs),
    },
    {
        .id = CALCDATA_AIR_STEP_MANIFOLD,
        .scope = CALCDATA_SCOPE_BANK,
        .process = air_manifold,
        .dependencies = air_manifold_dependencies,
        .dependencies_count = ITEMSOF(air_manifold_dependencies),
        .outputs = air_manifold_outputs,
        .outputs_count = ITEMSOF(air_manifold_outputs),
    },
    {
        .id = CALCDATA_AIR_STEP_MODEL,
        .scope = CALCDATA_SCOPE_BANK,
        .process = air_model,
        .configure = model_configure,
        .outputs = air_model_outputs,
        .outputs_count = ITEMSOF(air_model_outputs),
    },
    {
        .id = CALCDATA_AIR_STEP_CHARGE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = air_charge,
        .configure = charge_configure,
        .dependencies = air_charge_dependencies,
        .dependencies_count = ITEMSOF(air_charge_dependencies),
        .outputs = air_charge_outputs,
        .outputs_count = ITEMSOF(air_charge_outputs),
    },
    {
        .id = CALCDATA_AIR_STEP_BANK_MAF,
        .scope = CALCDATA_SCOPE_BANK,
        .process = air_bank_maf,
        .dependencies = air_bank_maf_dependencies,
        .dependencies_count = ITEMSOF(air_bank_maf_dependencies),
        .outputs = air_bank_maf_outputs,
        .outputs_count = ITEMSOF(air_bank_maf_outputs),
    },
    {
        .id = CALCDATA_AIR_STEP_TOTAL_MAF,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = air_total_maf,
        .configure = total_maf_configure,
        .outputs = air_total_maf_outputs,
        .outputs_count = ITEMSOF(air_total_maf_outputs),
    },
};

static const ecu_core_calcdata_node_t calcdata_node_air = {
    .id = CALCDATA_NODE_AIR,
    .steps = air_steps,
    .steps_count = ITEMSOF(air_steps),
};

static void air_alpha(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *type = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *charge = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *maf = step->inputs[2].value;
  ecu_core_runtime_value_ctx_t result = {0};
  const ecu_config_calcdata_setup_iat_sensor_t *sensor;

  if(type->valid && type->value >= 0 && type->value < ECU_CONFIG_IO_IAT_MAX) {
    sensor = &ctx->calibration->calcdata.setup.iat_model.sensors[(uint32_t)type->value];
    result = sensor->alpha_blending.model == CALCDATA_IAT_MODEL_MAF ? *maf : *charge;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

static void air_manifold(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *iat_value = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *type = step->inputs[1].value;
  const ecu_core_runtime_value_ctx_t *ect_value = step->inputs[2].value;
  const ecu_core_runtime_value_ctx_t *iat_alpha_blending = step->inputs[3].value;
  const ecu_core_runtime_value_ctx_t *period = step->inputs[4].value;
  ecu_core_runtime_banked_source_bank_iat_ctx_t *data_iat = &ctx->runtime.banked.source.banks[bank].data_iat;
  ecu_core_runtime_value_ctx_t output_value = *iat_value;
  float blending, blending_volume_sum, lpf_value;
  bool valid = false;
  const ecu_config_calcdata_setup_iat_sensor_t *iat_config;

  if(iat_value->valid && type->valid && type->value >= 0 && type->value < ECU_CONFIG_IO_IAT_MAX &&
      iat_alpha_blending->valid && ect_value->valid && period->valid && period->value > 0.0f) {
    iat_config = &ctx->calibration->calcdata.setup.iat_model.sensors[(uint32_t)type->value];

    blending = CLAMPF(iat_alpha_blending->value, 0.0f, 1.0f);
    valid = true;
    blending_volume_sum = 0;
    for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
        f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
      data_iat->blending[f].unfiltered = blending;
      blending_volume_sum += iat_config->alpha_blending.filters[f].volume;
    }
    if(blending_volume_sum > 0.0f) {
      blending_volume_sum = 1.0f / blending_volume_sum;
    } else {
      valid = false;
      data_iat->blending_valid = false;
      for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
          f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
        data_iat->blending[f].filtered = data_iat->blending[f].unfiltered;
      }
    }

    if(data_iat->blending_valid) {
      for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
          f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
        lpf_value = iat_config->alpha_blending.filters[f].low_pass;
        lpf_value *= 1000.0f / period->value;
        data_iat->blending[f].filtered = BLEND(data_iat->blending[f].filtered,
            data_iat->blending[f].unfiltered, lpf_value);
      }

      blending = 0.0f;
      for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
          f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
        blending += data_iat->blending[f].filtered * iat_config->alpha_blending.filters[f].volume * blending_volume_sum;
      }
    } else {
      for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
          f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
        data_iat->blending[f].filtered = data_iat->blending[f].unfiltered;
      }
    }

    output_value.value = BLEND(ect_value->value, iat_value->value, blending);
  }
  data_iat->blending_valid = valid;
  calcdata_step_publish(ctx, step, 0, output_value);
}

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
      model.value = i;
      model.valid = true;
      break;
    }
  }
  calcdata_step_publish(ctx, step, 0, ve);
  calcdata_step_publish(ctx, step, 1, model);
}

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
  const ecu_core_runtime_value_ctx_t *ve = step->inputs[step->inputs_count - 2].value;
  const ecu_core_runtime_value_ctx_t *model = step->inputs[step->inputs_count - 1].value;
  ecu_core_runtime_value_ctx_t result = {0};
  float pressure = setup->normal_conditions.absolute_pressure;
  float density = math_calc_air_density_mgcc(setup->normal_conditions.air_temperature, pressure);
  uint32_t input = 0;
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
  calcdata_step_publish(ctx, step, 0, result);
}

static void air_bank_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[0].value;
  const ecu_core_runtime_value_ctx_t *charge = step->inputs[1].value;
  ecu_core_runtime_value_ctx_t result = {0};
  uint32_t count = 0;

  for(uint32_t i = 0; i < ctx->runtime.global.cylinders_count; i++) {
    if(ctx->calibration->cylinders.cylinders[i].bank == bank) {
      count++;
    }
  }
  if(rpm->valid && charge->valid) {
    result.value = charge->value * (rpm->value * 0.5f) * count * 0.00006f;
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

static error_t total_maf_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_BANK,
          .bank = {
              .instance_mode = CALCDATA_INSTANCE_FIXED,
              .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
          }
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  error_t err = E_OK;

  do {
    for(ecu_bank_t i = 0; i < ctx->calibration->cylinders.banks_count; i++) {
      input.parameter.bank.instance = i;
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void air_total_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_value_ctx_t result = { .valid = true };

  for(uint32_t i = 0; i < step->inputs_count; i++) {
    result.value += step->inputs[i].value->value;
    result.valid &= step->inputs[i].value->valid;
  }
  calcdata_step_publish(ctx, step, 0, result);
}

error_t calcdata_air_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &calcdata_node_air;
  } while(0);

  return err;
}
