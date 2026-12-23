/*
 * calcdata_engine_idle_rpm.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_idle_rpm.h"
#include "EngineState/calcdata_engine_idle.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "EngineState/calcdata_engine_internal.h"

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

static const ecu_core_calcdata_dependency_t dependencies[] = {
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

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_IDLE_RPM_OUTPUT_RPM_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_idle_rpm,
    .configure = rpm_configure,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_IDLE_CHILD_RPM,
    .steps = &step_config,
    .steps_count = 1
};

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
  bool high = running && engine_internal(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG);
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
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_RPM_OUTPUT_RPM_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = speed,
      .valid = true
  });
}

error_t calcdata_engine_idle_rpm_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
