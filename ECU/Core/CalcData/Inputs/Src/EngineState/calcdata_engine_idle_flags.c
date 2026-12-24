/*
 * calcdata_engine_idle_flags.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_idle_flags.h"
#include "EngineState/calcdata_engine_idle.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_ENGINE_IDLE_FLAGS_STEP_POSITION = 0,
  CALCDATA_ENGINE_IDLE_FLAGS_STEP_RPM,
  CALCDATA_ENGINE_IDLE_FLAGS_STEP_COMBINE
}ecu_core_calcdata_engine_idle_flags_step_t;

typedef enum {
  CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_POS_IDLE_FLAG = 0,

  CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_MAX
}ecu_core_calcdata_engine_idle_position_output_t;

static error_t position_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void engine_idle_position(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t position_outputs[] = {
    [CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_POS_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
    },
};

typedef enum {
  CALCDATA_ENGINE_IDLE_RPM_INPUT_RUNUP_FLAG = 0,
  CALCDATA_ENGINE_IDLE_RPM_INPUT_RPM,

  CALCDATA_ENGINE_IDLE_RPM_INPUT_MAX
}ecu_core_calcdata_engine_idle_rpm_input_t;

typedef enum {
  CALCDATA_ENGINE_IDLE_RPM_OUTPUT_RPM_IDLE_FLAG = 0,

  CALCDATA_ENGINE_IDLE_RPM_OUTPUT_MAX
}ecu_core_calcdata_engine_idle_rpm_output_t;

typedef enum {
  CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_THRESHOLD_LOW = 0,
  CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_THRESHOLD_HIGH,

  CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_MAX
}ecu_core_calcdata_engine_idle_rpm_bank_input_t;

static error_t rpm_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void engine_idle_rpm(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t rpm_dependencies[] = {
    [CALCDATA_ENGINE_IDLE_RPM_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_IDLE_RPM_INPUT_RPM] = {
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
};

static const ecu_core_calcdata_parameter_ref_t rpm_outputs[] = {
    [CALCDATA_ENGINE_IDLE_RPM_OUTPUT_RPM_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG
    },
};

typedef enum {
  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RUNUP_FLAG = 0,
  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_POS_IDLE_FLAG,
  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RPM_IDLE_FLAG,

  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_MAX
}ecu_core_calcdata_engine_idle_flags_input_t;

typedef enum {
  CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_IDLE_FLAG = 0,
  CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_ECON_IDLE_FLAG,

  CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_MAX
}ecu_core_calcdata_engine_idle_flags_output_t;

static void engine_idle_flags(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t flags_dependencies[] = {
    [CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_IDLE_FLAGS_INPUT_POS_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RPM_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t flags_outputs[] = {
    [CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
    },
    [CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_ECON_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG
    },
};

static const ecu_core_calcdata_step_t steps[] = {
    {
        .id = CALCDATA_ENGINE_IDLE_FLAGS_STEP_POSITION,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_idle_position,
        .configure = position_configure,
        .outputs = position_outputs,
        .outputs_count = ITEMSOF(position_outputs)
    },
    {
        .id = CALCDATA_ENGINE_IDLE_FLAGS_STEP_RPM,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_idle_rpm,
        .configure = rpm_configure,
        .dependencies = rpm_dependencies,
        .dependencies_count = ITEMSOF(rpm_dependencies),
        .outputs = rpm_outputs,
        .outputs_count = ITEMSOF(rpm_outputs)
    },
    {
        .id = CALCDATA_ENGINE_IDLE_FLAGS_STEP_COMBINE,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = engine_idle_flags,
        .dependencies = flags_dependencies,
        .dependencies_count = ITEMSOF(flags_dependencies),
        .outputs = flags_outputs,
        .outputs_count = ITEMSOF(flags_outputs)
    }
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_IDLE_CHILD_FLAGS,
    .steps = steps,
    .steps_count = ITEMSOF(steps)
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
  float limit = ctx->runtime.state.global.idle_position ? idle->pos_flag_thr_h : idle->pos_flag_thr_l;
  bool position = step->inputs_count > 0;
  const ecu_core_runtime_value_ctx_t *input;

  for(uint32_t i = 0; i < step->inputs_count; i++) {
    input = step->inputs[i].value;
    position &= input->valid && input->value <= limit;
  }
  ctx->runtime.state.global.idle_position = position;
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_POSITION_OUTPUT_POS_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = position,
      .valid = true
  });
}

static error_t rpm_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t inputs[] = {
      [CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_THRESHOLD_LOW] = {
          .parameter = {
              .address = CALCDATA_ADDRESS_BANK,
              .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_L
          },
          .time = CALCDATA_DEPENDENCY_CURRENT
      },
      [CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_THRESHOLD_HIGH] = {
          .parameter = {
              .address = CALCDATA_ADDRESS_BANK,
              .bank.parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_RPM_THR_FLAG_H
          },
          .time = CALCDATA_DEPENDENCY_CURRENT
      }
  };
  error_t err = E_OK;

  do {
    for(ecu_bank_t bank = 0; bank < ctx->calibration->cylinders.banks_count; bank++) {
      for(uint32_t i = 0; i < ITEMSOF(inputs); i++) {
        inputs[i].parameter.bank.instance = bank;
        err = calcdata_builder_input(builder, &inputs[i]);
        BREAK_IF(err != E_OK);
      }
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void engine_idle_rpm(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[CALCDATA_ENGINE_IDLE_RPM_INPUT_RPM].value;
  bool running = ecu_get_value_safe(step->inputs[CALCDATA_ENGINE_IDLE_RPM_INPUT_RUNUP_FLAG].value, 0);
  bool high = running && ctx->runtime.state.global.idle_rpm;
  bool speed = rpm->valid;
  ecu_core_calcdata_engine_idle_rpm_bank_input_t selection = high ?
      CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_THRESHOLD_HIGH : CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_THRESHOLD_LOW;
  uint32_t offset;
  const ecu_core_runtime_value_ctx_t *threshold;

  for(uint32_t i = 0; i < ctx->runtime.global.banks_count; i++) {
    offset = CALCDATA_ENGINE_IDLE_RPM_INPUT_MAX + i * CALCDATA_ENGINE_IDLE_RPM_BANK_INPUT_MAX;
    threshold = step->inputs[offset + selection].value;
    speed &= threshold->valid && rpm->value <= threshold->value;
  }
  ctx->runtime.state.global.idle_rpm = speed;
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_RPM_OUTPUT_RPM_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = speed,
      .valid = true
  });
}

static void engine_idle_flags(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_ENGINE_IDLE_FLAGS_INPUT_POS_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *speed = step->inputs[CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RPM_IDLE_FLAG].value;
  bool idle = ecu_get_value_safe(runup, 0) && ecu_get_value_safe(position, 0);
  bool low = ecu_get_value_safe(speed, 0);

  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = idle && low,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_ECON_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = idle && !low,
      .valid = true
  });
}

error_t calcdata_engine_idle_flags_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
