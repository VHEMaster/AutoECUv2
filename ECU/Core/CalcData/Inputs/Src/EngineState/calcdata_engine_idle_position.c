/*
 * calcdata_engine_idle_position.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_idle_position.h"
#include "EngineState/calcdata_engine_idle.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "EngineState/calcdata_engine_internal.h"

typedef enum {
  CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_POS_IDLE_FLAG = 0,

  CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_MAX
}ecu_core_calcdata_engine_idle_position_output_t;

static error_t position_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void engine_idle_position(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_POS_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_idle_position,
    .configure = position_configure,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_IDLE_CHILD_POSITION,
    .steps = &step_config,
    .steps_count = 1
};

static error_t position_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_BANK,
          .bank.instance_mode = CALCDATA_INSTANCE_FIXED
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  error_t err = E_OK;
  uint32_t count = ctx->calibration->cylinders.banks_count;

  do {
    switch(ctx->calibration->calcdata.setup.idle.pos_flag_mode) {
      case CALCDATA_IDLE_POS_FLAG_MODE_APS:
        input.parameter.address = CALCDATA_ADDRESS_GLOBAL;
        input.parameter.global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION;
        count = 1;
        break;
      case CALCDATA_IDLE_POS_FLAG_MODE_MAP:
        input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE;
        break;
      case CALCDATA_IDLE_POS_FLAG_MODE_TPS:
        input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION;
        break;
      case CALCDATA_IDLE_POS_FLAG_MODE_MAF:
        input.parameter.bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_MAF_MASSAIRFLOW;
        break;
      case CALCDATA_IDLE_POS_FLAG_MODE_NONE:
        count = 0;
        break;
      default:
        err = E_PARAM;
        break;
    }
    BREAK_IF(err != E_OK);

    for(ecu_bank_t bank = 0; bank < count; bank++) {
      if(input.parameter.address == CALCDATA_ADDRESS_BANK) {
        input.parameter.bank.instance = bank;
      }
      err = calcdata_builder_input(builder, &input);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void engine_idle_position(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  float limit = engine_internal(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG) ? idle->pos_flag_thr_h : idle->pos_flag_thr_l;
  bool position = step->inputs_count > 0;
  const ecu_core_runtime_value_ctx_t *input;

  for(uint32_t i = 0; i < step->inputs_count; i++) {
    input = step->inputs[i].value;
    position &= input->valid && input->value <= limit;
  }
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_POS_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = position,
      .valid = true
  });
}

error_t calcdata_engine_idle_position_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
