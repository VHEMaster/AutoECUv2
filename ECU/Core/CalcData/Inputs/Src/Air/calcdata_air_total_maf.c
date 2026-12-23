/*
 * calcdata_air_total_maf.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Air/calcdata_air_total_maf.h"
#include "Air/calcdata_air.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "math_misc.h"

typedef enum {
  CALCDATA_AIR_TOTAL_MAF_OUTPUT_MASS_AIR_FLOW = 0,

  CALCDATA_AIR_TOTAL_MAF_OUTPUT_MAX
}ecu_core_calcdata_air_total_maf_output_t;

static error_t total_maf_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void air_total_maf(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_AIR_TOTAL_MAF_OUTPUT_MASS_AIR_FLOW] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = air_total_maf,
    .configure = total_maf_configure,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_AIR_CHILD_TOTAL_MAF,
    .steps = &step_config,
    .steps_count = 1
};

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
  calcdata_step_publish(ctx, step, CALCDATA_AIR_TOTAL_MAF_OUTPUT_MASS_AIR_FLOW, result);
}

error_t calcdata_air_total_maf_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
