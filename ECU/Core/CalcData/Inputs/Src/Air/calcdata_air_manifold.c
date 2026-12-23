/*
 * calcdata_air_manifold.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air_manifold.h"
#include "Air/calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_MANIFOLD_INPUT_IAT_TEMPERATURE = 0,
  CALCDATA_AIR_MANIFOLD_INPUT_IAT_TYPE,
  CALCDATA_AIR_MANIFOLD_INPUT_ECT_TEMPERATURE,
  CALCDATA_AIR_MANIFOLD_INPUT_IAT_ALPHA_BLENDING,
  CALCDATA_AIR_MANIFOLD_INPUT_PERIOD,

  CALCDATA_AIR_MANIFOLD_INPUT_MAX
}ecu_core_calcdata_air_manifold_input_t;

typedef enum {
  CALCDATA_AIR_MANIFOLD_OUTPUT_IAT_MANIFOLD = 0,

  CALCDATA_AIR_MANIFOLD_OUTPUT_MAX
}ecu_core_calcdata_air_manifold_output_t;

static void air_manifold(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_AIR_MANIFOLD_INPUT_IAT_TEMPERATURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TEMPERATURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_MANIFOLD_INPUT_IAT_TYPE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TYPE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_MANIFOLD_INPUT_ECT_TEMPERATURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_MANIFOLD_INPUT_IAT_ALPHA_BLENDING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_ALPHA_BLENDING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_AIR_MANIFOLD_INPUT_PERIOD] = {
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

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_AIR_MANIFOLD_OUTPUT_IAT_MANIFOLD] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = air_manifold,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_AIR_CHILD_MANIFOLD,
    .steps = &step_config,
    .steps_count = 1
};

static void air_manifold(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *iat_value = step->inputs[CALCDATA_AIR_MANIFOLD_INPUT_IAT_TEMPERATURE].value;
  const ecu_core_runtime_value_ctx_t *type = step->inputs[CALCDATA_AIR_MANIFOLD_INPUT_IAT_TYPE].value;
  const ecu_core_runtime_value_ctx_t *ect_value = step->inputs[CALCDATA_AIR_MANIFOLD_INPUT_ECT_TEMPERATURE].value;
  const ecu_core_runtime_value_ctx_t *iat_alpha_blending = step->inputs[CALCDATA_AIR_MANIFOLD_INPUT_IAT_ALPHA_BLENDING].value;
  const ecu_core_runtime_value_ctx_t *period = step->inputs[CALCDATA_AIR_MANIFOLD_INPUT_PERIOD].value;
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
  calcdata_step_publish(ctx, step, CALCDATA_AIR_MANIFOLD_OUTPUT_IAT_MANIFOLD, output_value);
}

error_t calcdata_air_manifold_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
