/*
 * calcdata_air_bank_maf.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air_bank_maf.h"
#include "Air/calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_BANK_MAF_INPUT_RPM = 0,
  CALCDATA_AIR_BANK_MAF_INPUT_CYCLE_CHARGE,

  CALCDATA_AIR_BANK_MAF_INPUT_MAX
}ecu_core_calcdata_air_bank_maf_input_t;

typedef enum {
  CALCDATA_AIR_BANK_MAF_OUTPUT_MASS_AIR_FLOW = 0,

  CALCDATA_AIR_BANK_MAF_OUTPUT_MAX
}ecu_core_calcdata_air_bank_maf_output_t;

static void air_bank_maf(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_AIR_BANK_MAF_INPUT_RPM] = {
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
    [CALCDATA_AIR_BANK_MAF_INPUT_CYCLE_CHARGE] = {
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

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_AIR_BANK_MAF_OUTPUT_MASS_AIR_FLOW] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = air_bank_maf,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_AIR_CHILD_BANK_MAF,
    .steps = &step_config,
    .steps_count = 1
};

static void air_bank_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[CALCDATA_AIR_BANK_MAF_INPUT_RPM].value;
  const ecu_core_runtime_value_ctx_t *charge = step->inputs[CALCDATA_AIR_BANK_MAF_INPUT_CYCLE_CHARGE].value;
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
  calcdata_step_publish(ctx, step, CALCDATA_AIR_BANK_MAF_OUTPUT_MASS_AIR_FLOW, result);
}

error_t calcdata_air_bank_maf_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
