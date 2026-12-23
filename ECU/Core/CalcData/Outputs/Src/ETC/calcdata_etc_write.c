/*
 * calcdata_etc_write.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "ETC/calcdata_etc_write.h"
#include "ETC/calcdata_etc.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "ETC/calcdata_etc_channel.h"

static error_t etc_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void etc_write(ecu_core_ctx_t *ctx, const void *userdata);

static const uint32_t etc_parameters[] = {
    ECU_MODULE_ETC_WRITE_PARAM_ENABLED,
    ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET,
    ECU_MODULE_ETC_WRITE_PARAM_AREA_TARGET,
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = etc_write,
    .configure = etc_write_configure
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ETC_CHILD_WRITE,
    .steps = &step_config,
    .steps_count = 1
};

static error_t etc_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_BANK,
          .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_POSITION
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_MODULE,
          .type = ECU_MODULE_TYPE_ETC,
          .read_write = ECU_COMMON_WRITE
      }
  };
  error_t err = E_OK;

  do {
    for(ecu_bank_t bank = 0; bank < ctx->calibration->cylinders.banks_count; bank++) {
      input.parameter.bank.instance = bank;
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
    BREAK_IF(err != E_OK);

    for(uint32_t i = 0; i < ECU_MODULE_ETC_MAX; i++) {
      output.direct.bitfield.instance = i;
      for(uint32_t j = 0; j < ITEMSOF(etc_parameters); j++) {
        output.direct.bitfield.parameter = etc_parameters[j];
        err = calcdata_builder_output(builder, &output);
        BREAK_IF(err != E_OK);
      }
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void etc_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_global_parameters_ctx_t *internal = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL];
  ecu_core_runtime_value_ctx_t *params;
  uint32_t count;
  float sum;

  for(uint32_t i = 0; i < ECU_MODULE_ETC_MAX; i++) {
    params = internal->modules[ECU_MODULE_TYPE_ETC][i].params[ECU_COMMON_WRITE];
    count = 0;
    sum = 0.0f;

    for(ecu_bank_t bank = 0; bank < step->inputs_count; bank++) {
      if(etc_channel(ctx, bank) == i && step->inputs[bank].value->valid) {
        sum += step->inputs[bank].value->value;
        count++;
      }
    }
    params[ECU_MODULE_ETC_WRITE_PARAM_ENABLED].value = count > 0;
    params[ECU_MODULE_ETC_WRITE_PARAM_ENABLED].valid = true;
    params[ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET].valid = count > 0;
    params[ECU_MODULE_ETC_WRITE_PARAM_POS_TARGET].value = count ? sum / count : 0.0f;
    params[ECU_MODULE_ETC_WRITE_PARAM_AREA_TARGET].valid = false;
  }
}

error_t calcdata_etc_write_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
